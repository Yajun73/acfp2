<?php
	error_reporting(0);
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{
		case "Download Start":
			$ret = ppython("msadl::upgrade",'start');
			
			echo $ret;	
			break;
		case "Download":

			$fileName = $_FILES['downloadfile']['name'];
			
			

			move_uploaded_file($_FILES["downloadfile"]["tmp_name"],
			"../../" . $_FILES["downloadfile"]["name"]);
			
			//echo "Stored in: /" . $fileName . "," . $fileSize . "," . $fileType;
			try {
				$filepath = "../" . $fileName;
				
				
				$ret = ppython("msadl::upgrade",'download',$filepath);
				
				echo $ret;
			} catch (Exception $e) {
				echo $e->getMessage();
			}

		
			break;
		case "Download Complete":
			$ret = ppython("msadl::upgrade",'dl_complete');
			
			echo $ret;	
			break;
		case "Upgrade":

			$fileName = $_FILES['downloadfile']['name'];
			
			

			move_uploaded_file($_FILES["downloadfile"]["tmp_name"],
			"../../" . $_FILES["downloadfile"]["name"]);
			
			//echo "Stored in: /" . $fileName . "," . $fileSize . "," . $fileType;
			try {
				$filepath = "../" . $fileName;
				
				
				$ret = ppython("msadl::upgrade",'upgrade',$filepath);
				echo $ret;
			} catch (Exception $e) {
				echo $e->getMessage();
			}

		
			break;
		case "Run A":
			
			$image 		= "ImageA";
			$ret = ppython("msadl::upgrade",'run','.bin',$image);
			
			echo $ret;		
			
			break;
		case "Run B":
			
			$image 		= "ImageB";
			$ret = ppython("msadl::upgrade",'run','.bin',$image);
			
			echo $ret;		
			
			break;
		
		case "Commit A":
			$image 		= "ImageA";
			$ret = ppython("msadl::upgrade",'commit','.bin',$image);
			
			echo $ret;		
			
			break;
		case "Commit B":
			$image 		= "ImageB";
			$ret = ppython("msadl::upgrade",'commit','.bin',$image);
			
			echo $ret;		
			
			break;
		case "Get Status":
			$ret = ppython("msadl::upgrade_status");
			
			echo json_encode($ret);		
			
			break;
		case "Get Current Image":
			$ret = ppython("msadl::ReadCurrentImage");
			
			echo $ret;		
			
			break;
		case "Package":


			// $mainfilefileName = $_FILES['mainfile']['name'] + ".1";
			// $abcfileName = $_FILES['abcfile']['name'] + ".2";

			$mainfilefileName = md5(implode($_FILES['mainfile'], '')) . '.bin';
			$abcfileName = md5(implode($_FILES['abcfile'], '')) . '.bin';

			// echo $mainfilefileName. '----' . $abcfileName;
			// exit;

			// $fileSize = ($_FILES["dlfile"]["size"] / 1024) . " Kb";
			$fileType=  $_FILES["mainfile"]["type"];
			if ($_FILES["mainfile"]["error"] > 0)
			{
				echo "Return Code xxxx: " . $_FILES["mainfile"]["error"];
			}
			else
			{
				// if (file_exists("../../" . $_FILES["dlfile"]["name"]))
				// {
				// 	echo $fileName . " already exists. ";
				// }
				// else
				// {
					// move_uploaded_file($_FILES["mainfile"]["tmp_name"],
					// "../../" . $_FILES["mainfile"]["name"]);
					// move_uploaded_file($_FILES["abcfile"]["tmp_name"],
					// "../../" . $_FILES["abcfile"]["name"]);
					
					move_uploaded_file($_FILES["mainfile"]["tmp_name"],
					"../../" . $mainfilefileName);
					move_uploaded_file($_FILES["abcfile"]["tmp_name"],
					"../../" . $abcfileName);

					//echo "Stored in: /" . $fileName . "," . $fileSize . "," . $fileType;
					try {
						$mainfile = "../" . $mainfilefileName;
						$abcfile = "../" . $abcfileName;
						
						$ret = ppython("msadl::package",$mainfile,$abcfile);
						echo $ret;	
					} catch (Exception $e) {
						echo $e->getMessage();
					}
				//}

			}
					
			
			break;
		
		default:
			echo "null";
	}



?>