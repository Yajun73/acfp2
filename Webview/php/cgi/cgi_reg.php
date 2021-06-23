<?php
	require_once("../php_python.php"); 
	$str = "Test, php invoke python ok!";
	// $arrayName = array('aaa' => 'vaaa', 'bbb' => 'vbbb', 'ccc' => 'vccc' );
	// echo json_encode($arrayName);
	$opt = $_GET['opt'];
	#$ret = ppython("hello::echo", $str);
	// $ret = ppython("gpio::get_gpio_main");
	// echo $ret;

	switch ($opt)
	{
		case "get_reg":
			$reg = $_GET['reg'];
			$ret = ppython("reg::get_reg", $reg);
			echo json_encode($ret);
		  	break;

		case "set_reg":
			$reg 	= $_POST['reg'];
			$idx 	= $_POST['idx'];
			$val 	= $_POST['val'];
			$ret = ppython("reg::set_reg", $reg, $idx, $val);
			echo $ret;
		  	break;

		case "get_regmap":
			$reg = $_GET['reg'];
			$ret = ppython("reg::get_regmap", $reg);
			echo $ret;
		  	break;


		case "get_regval":
			$reg_val = $_GET['reg_val'];
			$ret = ppython("reg::get_regval", $reg_val);
			echo $ret;
		  	break;

		// case "checksum_all_and_tag":
		// 	$p1 = $_GET['p1'];
		// 	$p2 = $_GET['p2'];
		// 	$p3 = $_GET['p3'];
		// 	$p4 = $_GET['p4'];
		// 	$ret = ppython("reg::checksum_all_and_tag", $p1, $p2, $p3, $p4);
		// 	echo json_encode($ret);
		//   	break;

		case "get_regval_one":
			$reg_addr = $_GET['reg_addr'];
			$ret = ppython("reg::get_regval_one", $reg_addr);
			echo json_encode($ret);
		  	break;

		case "set_regval_one":
			$reg_addr = $_GET['reg_addr'];
			$reg_val  = $_GET['reg_val'];
			$ret = ppython("reg::set_regval_one", $reg_addr, $reg_val);
			echo $ret;
		  	break;

		case "set_dlfiles":
			$fileName = $_FILES['dlfile']['name'];
			$fileSize = ($_FILES["dlfile"]["size"] / 1024) . " Kb";
			$fileType=  $_FILES["dlfile"]["type"];

			// if ($_FILES["dlfile"]["type"] == "application/octet-stream")
			// {
				if ($_FILES["dlfile"]["error"] > 0)
				{
					echo "Return Code ****: " . $_FILES["dlfile"]["error"];
				}
				else
				{
					// if (file_exists("../../" . $_FILES["dlfile"]["name"]))
					// {
					// 	echo $fileName . " already exists. ";
					// }
					// else
					// {
						move_uploaded_file($_FILES["dlfile"]["tmp_name"],
						"../../" . $_FILES["dlfile"]["name"]);

						//echo "Stored in: /" . $fileName . "," . $fileSize . "," . $fileType;
						try {
							$dlfilespath = "../" . $fileName;
							$ret = ppython("reg::set_dlfiles",$dlfilespath);
							// echo $ret;
							echo json_encode($ret);
						} catch (Exception $e) {
							echo $e->getMessage();
						}
					//}

				}
			// }
			// else
			// {
			// 	;//echo " ";
			// }
			break;

		case "get_flash":
			$reg = $_GET['reg'];
			$ret = ppython("reg::get_flash", $reg);
			echo $ret;
		  	break;


		default:
			echo "null";
	}

	//echo "100110";
?>