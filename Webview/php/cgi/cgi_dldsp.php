<?php
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{
		case "set_dldsp":
			$fileName = $_FILES['binfile']['name'];
			$fileSize = ($_FILES["binfile"]["size"] / 1024) . " Kb";
			$fileType=  $_FILES["binfile"]["type"];
			
			if ($_FILES["binfile"]["type"] == "application/octet-stream")
			{
				if ($_FILES["binfile"]["error"] > 0)
				{
					echo "Return Code: " . $_FILES["binfile"]["error"];
				}
				else
				{
					if (file_exists("../../" . $_FILES["binfile"]["name"]))
					{
						echo $fileName . " already exists. ";
					}
					else
					{
						move_uploaded_file($_FILES["binfile"]["tmp_name"],
						"../../" . $_FILES["binfile"]["name"]);
						//echo "Stored in: /" . $fileName . "," . $fileSize . "," . $fileType;
						$binfilepath = "../" . $fileName;
						$ret = ppython("dldsp::set_dldsp", $binfilepath);
						echo $ret;
					}
				}
			}
			else
			{
				echo "Invalid file";
			}
			break;

	case "set_package":
			$prod_type 		= $_GET['prod_type'];
			// $prod_version 	= $_GET['prod_version'];

			$bin_mfw_file_flag = 0;
			$bin_config_file_flag = 0;
			$bin_dsp_file_flag = 0;

			$up_files = '';

			$bin_config_Name = $_FILES['bin_config_file']['name'];
			$bin_config_Size = ($_FILES["bin_config_file"]["size"] / 1024) . " Kb";
			$bin_config_Type=  $_FILES["bin_config_file"]["type"];

			if ($_FILES["bin_config_file"]["type"] == "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet")
			{
				if ($_FILES["bin_config_file"]["error"] > 0)
				{
					echo "Return Code: " . $_FILES["bin_config_file"]["error"];
				}
				else
				{
					move_uploaded_file($_FILES["bin_config_file"]["tmp_name"], "../../".$bin_config_Name);
					//$bin_config_filepath = "../" . $bin_config_Name;
					//$ret = ppython("dldsp::set_package", $bin_config_Name);
					//echo $prod_type. "/" . $prod_version . $ret;
					$up_files = $up_files . $bin_config_Name . ',';
				}
			}
			else
			{
				;//echo " ";
			}

			$bin_dsp_Name = $_FILES['bin_dsp_file']['name'];
			$bin_dsp_Size = ($_FILES["bin_dsp_file"]["size"] / 1024) . " Kb";
			$bin_dsp_Type=  $_FILES["bin_dsp_file"]["type"];
			if ($_FILES["bin_dsp_file"]["type"] == "application/octet-stream")
			{
				if ($_FILES["bin_dsp_file"]["error"] > 0)
				{
					echo "Return Code: " . $_FILES["bin_dsp_file"]["error"];
				}
				else
				{
					move_uploaded_file($_FILES["bin_dsp_file"]["tmp_name"],"../../".$bin_dsp_Name);
					//$bin_dsp_filepath = "../" . $bin_dsp_Name;
					//$ret = ppython("dldsp::set_package", $bin_dsp_Name);
					//echo $ret;
					$up_files = $up_files . $bin_dsp_Name . ',';
				}
			}
			else
			{
				;//echo " ";
			}

			//Module Firmware: master and slave. 1 & 2
			$bin_mfw1_Name = $_FILES['bin_mfw_file1']['name'];
			$bin_mfw1_Size = ($_FILES["bin_mfw_file1"]["size"] / 1024) . " Kb";
			$bin_mfw1_Type=  $_FILES["bin_mfw_file1"]["type"];
			if ($_FILES["bin_mfw_file1"]["type"] == "application/octet-stream")
			{
				if ($_FILES["bin_mfw_file1"]["error"] > 0)
				{
					echo "Return Code: " . $_FILES["bin_mfw_file1"]["error"];
				}
				else
				{
					move_uploaded_file($_FILES["bin_mfw_file1"]["tmp_name"], "../../".$bin_mfw1_Name);
					//$bin_mfw1_filepath = "../" . $bin_mfw1_Name;
					//$ret = ppython("dldsp::set_package", $bin_mfw1_Name);
					//echo $ret;
					$up_files = $up_files . $bin_mfw1_Name . ',';
				}
			}
			else
			{
				;//echo " ";
			}

			$bin_mfw2_Name = $_FILES['bin_mfw_file2']['name'];
			$bin_mfw2_Size = ($_FILES["bin_mfw_file2"]["size"] / 1024) . " Kb";
			$bin_mfw2_Type=  $_FILES["bin_mfw_file2"]["type"];
			if ($_FILES["bin_mfw_file2"]["type"] == "application/octet-stream")
			{
				if ($_FILES["bin_mfw_file2"]["error"] > 0)
				{
					echo "Return Code: " . $_FILES["bin_mfw_file2"]["error"];
				}
				else
				{
					move_uploaded_file($_FILES["bin_mfw_file2"]["tmp_name"], "../../".$bin_mfw2_Name);
					//$bin_mfw2_filepath = "../" . $bin_mfw2_Name;
					//$ret = ppython("dldsp::set_package", $bin_mfw2_Name);
					//echo $ret;
					$up_files = $up_files . $bin_mfw2_Name . ',';
				}
			}
			else
			{
				;//echo " ";
			}

			echo $up_files;
			break;

		case "merge_files":
			$up_files = $_GET['up_files'];
			$prod_type = $_GET['prod_type'];
			// $prod_version = $_GET['prod_version'];
			$ret = ppython("dldsp::merge_files", $up_files, $prod_type);
			echo $ret;
			break;

		default:
			echo "null";
	}

?>